.DEFAULT_GOAL := help

CONTAINER_CMD ?= $(shell command -v podman >/dev/null 2>&1 && echo podman || echo docker)
CONTAINER_NAME = superbible4

# Extra flags for every container `run`. Auto-set when running nested inside a runClaudeInContainer sandbox
# (NESTED_PODMAN=1 makes --cgroups=disabled apply); empty on a normal host. On `run` lines only, never `build`.
# Only where the cgroup tree is read-only (an older host stack); elsewhere a nested run keeps
# its cgroup, so --memory, --cpus, --pids-limit and podman stats work.
PODMAN_RUN_FLAGS ?= $(if $(filter 1,$(NESTED_PODMAN)),$(if $(shell test -w /sys/fs/cgroup/cgroup.subtree_control || echo ro),--cgroups=disabled))

# The whole repo is mounted at /superbible4, so a script under any path resolves.
REPO_MOUNT = /superbible4
# The maintainer's tmux, git and gpg configuration, mounted when present (a symlinked dotfile by its real path). :Z relabels the host
# files for SELinux, as in the other projects of this template.
TMUX_FILE := $(HOME)/.tmux.conf
TMUX_REAL_PATH := $(shell readlink -f $(TMUX_FILE))
TMUX_MOUNT := $(shell if [ -f $(TMUX_REAL_PATH) ]; then echo "-v $(TMUX_REAL_PATH):/root/.tmux.conf:Z" ; fi)

GITCONFIG_FILE := $(HOME)/.gitconfig
GITCONFIG_REAL_PATH := $(shell readlink -f $(GITCONFIG_FILE))
GITCONFIG_MOUNT := $(shell if [ -f $(GITCONFIG_REAL_PATH) ]; then echo "-v $(GITCONFIG_REAL_PATH):/root/.gitconfig:Z" ; fi)

FILES_TO_MOUNT = -v $(shell pwd):$(REPO_MOUNT)/:Z \
                 -v ./entrypoint/shell.sh:/usr/local/bin/shell.sh:Z \
                 -v ./entrypoint/format.sh:/usr/local/bin/format.sh:Z \
                 $(TMUX_MOUNT) \
                 $(GITCONFIG_MOUNT)

# The demos open a window: pass the host display through for `make shell` and `make run`.
# An X11 or XWayland server refuses clients that lack its authority file ("Authorization required"), so XAUTHORITY is passed
# through and the file mounted when it exists.
XAUTH_FLAGS := $(if $(XAUTHORITY),$(shell [ -f "$(XAUTHORITY)" ] && echo '-e XAUTHORITY=$(XAUTHORITY) -v $(XAUTHORITY):$(XAUTHORITY):ro'))
USE_X = -e DISPLAY=$(DISPLAY) \
	$(XAUTH_FLAGS) \
	-v /tmp/.X11-unix:/tmp/.X11-unix \
	--security-opt label=type:container_runtime_t
# GPU render node for hardware GL (Wayland EGL / X11); skipped if /dev/dri is absent.
DRI_DEVICE := $(shell [ -d /dev/dri ] && echo "--device /dev/dri")
# Wayland for the Python demos. PyPI glfw ships an X11-only and a Wayland-only build and picks one from XDG_SESSION_TYPE
# (unset in the container, so it chose X11 and died with "Failed to open display"). The Wayland-only build lacks
# `glfwGetX11Window`, which imgui_bundle needs, and both bind the soname `libglfw.so.3`. So PYGLFW_LIBRARY points PyPI glfw at
# the Fedora system libglfw, a dual X11 + Wayland build (the `glfw` rpm); GLFW then picks Wayland at runtime from WAYLAND_DISPLAY.
#
# The host's Wayland socket, by itself, in a runtime directory of the container's own.  Never
# the host's whole XDG_RUNTIME_DIR: it also holds the ssh and gpg agents' sockets.  realpath
# follows WSL's link into /mnt/wslg, and is empty when there is no socket; programs then use X11.
CONTAINER_RUNTIME_DIR := /run/user/0
host_socket = $(if $(and $(XDG_RUNTIME_DIR),$(1)),$(realpath $(XDG_RUNTIME_DIR)/$(1)))
WAYLAND_SOCKET := $(call host_socket,$(WAYLAND_DISPLAY))
WAYLAND_FLAGS_FOR_CONTAINER = -e XDG_RUNTIME_DIR=$(CONTAINER_RUNTIME_DIR) \
	--tmpfs $(CONTAINER_RUNTIME_DIR):rw,mode=0700 \
	-e PYGLFW_LIBRARY=/usr/lib64/libglfw.so.3 \
	$(if $(WAYLAND_SOCKET),-e XDG_SESSION_TYPE=wayland -e WAYLAND_DISPLAY=wayland-0 -v $(WAYLAND_SOCKET):$(CONTAINER_RUNTIME_DIR)/wayland-0) \
	$(DRI_DEVICE)

# shell / shell-exec share ONE run invocation so the two cannot drift. shell is interactive; shell-exec
# runs a script or command with no TTY.
SHELL_RUN_FLAGS = --entrypoint /bin/bash \
	$(FILES_TO_MOUNT) \
	$(USE_X) \
	$(WAYLAND_FLAGS_FOR_CONTAINER)
SHELL_EXEC_ARGS = -c 'cd $(REPO_MOUNT) && $(if $(CMD),$(CMD),exec bash $(SCRIPT))'

.PHONY: all
all: shell ## Build the image and get a shell in it

.PHONY: image
image: ## Build the podman image (toolchain, GLUT/GL headers, Xvfb; the source is bind-mounted, never baked)
	$(CONTAINER_CMD) build -t $(CONTAINER_NAME) .

.PHONY: shell
shell: image ## Get a shell in an ephemeral container (X11 + Wayland passthrough)
	$(CONTAINER_CMD) run -it --rm $(PODMAN_RUN_FLAGS) \
		$(SHELL_RUN_FLAGS) \
		$(CONTAINER_NAME) \
		/usr/local/bin/shell.sh

.PHONY: shell-exec
# shell-exec depends on image (NOT format) so a batch run never reformats the source.
# First line of a target that runs in the image and must not build it: say what to run
# when the image is absent.
REQUIRE_IMAGE = @$(CONTAINER_CMD) image exists $(CONTAINER_NAME) || \
	{ echo "no '$(CONTAINER_NAME)' image: run 'make image' first"; exit 2; }

shell-exec: ## Run a script/command in the container env (no TTY): make shell-exec SCRIPT=path | CMD='...'
	$(if $(strip $(SCRIPT)$(CMD)),,$(error usage: make shell-exec SCRIPT=<repo path> | CMD="..."))
	$(REQUIRE_IMAGE)
	$(CONTAINER_CMD) run --rm $(PODMAN_RUN_FLAGS) \
		$(SHELL_RUN_FLAGS) \
		$(CONTAINER_NAME) \
		/usr/local/bin/shell.sh $(SHELL_EXEC_ARGS)

.PHONY: format
format: image ## Format the first-party C/C++ (clang-format) and the Python port (ruff) in the container
	$(CONTAINER_CMD) run --rm $(PODMAN_RUN_FLAGS) \
		--entrypoint /bin/bash \
		$(FILES_TO_MOUNT) \
		$(CONTAINER_NAME) \
		/usr/local/bin/format.sh
	$(MAKE) format-markdown

# For CI: format, then fail if that changed a tracked file. It compares with the index, so stage your edits first.
.PHONY: check-format
check-format: format ## Fail if `make format` would change a file (stage your edits first)
	git diff --exit-code

# The Python port (python/) and the C++ demos run from one image. The Python demos use PyOpenGL and GLFW and run on
# Wayland or X11. run-c starts a C++ demo on X11 (or XWayland) through the system freeglut, an X11 build; GLUT=glfw
# builds it with the GLUT shim on GLFW instead, which opens a native Wayland window on a Wayland session.
.PHONY: run
run: image ## Run a Python demo on your display: make run DEMO=chapt01/block
	@[ -n "$(DEMO)" ] || { echo 'usage: make run DEMO=<chapter>/<demo> (make list shows them)'; exit 2; }
	$(CONTAINER_CMD) run -it --rm $(PODMAN_RUN_FLAGS) \
		$(SHELL_RUN_FLAGS) \
		$(CONTAINER_NAME) \
		/usr/local/bin/shell.sh -c 'cd $(REPO_MOUNT) && exec tools/run_python_demo.sh $(DEMO)'

.PHONY: run-c
run-c: image ## Build and run a C++ demo: make run-c DEMO=chapt01/block [GLUT=glfw for native Wayland]
	@[ -n "$(DEMO)" ] || { echo 'usage: make run-c DEMO=<chapter>/<demo> [GLUT=glfw]'; exit 2; }
	$(CONTAINER_CMD) run -it --rm $(PODMAN_RUN_FLAGS) \
		$(SHELL_RUN_FLAGS) \
		$(CONTAINER_NAME) \
		/usr/local/bin/shell.sh -c 'cd $(REPO_MOUNT) && GLUT=$(or $(GLUT),freeglut) exec tools/run_c_demo.sh $(DEMO)'

.PHONY: list
list: ## List the demos that have a Python port
	@cd python && find chapt* -mindepth 1 -maxdepth 1 -type d ! -name __pycache__ | sort

.PHONY: check
check: image ## Import every module of the Python port (no display)
	$(CONTAINER_CMD) run --rm $(PODMAN_RUN_FLAGS) \
		--entrypoint /bin/bash \
		$(FILES_TO_MOUNT) \
		$(CONTAINER_NAME) \
		/usr/local/bin/shell.sh -c 'cd $(REPO_MOUNT) && exec python tools/check_python_imports.py'

# In build/ci-<glut>, apart from the other targets' build directories.
.PHONY: build-c
build-c: image ## Compile every C++ demo, with freeglut and then with the GLUT shim on GLFW
	$(CONTAINER_CMD) run --rm $(PODMAN_RUN_FLAGS) \
		--entrypoint /bin/bash \
		$(FILES_TO_MOUNT) \
		$(CONTAINER_NAME) \
		$(REPO_MOUNT)/tools/build_c_demos.sh

# The two gates of the C++ demos. The build directories are under build/ (gitignored); an image without clang's
# sanitizer runtime (compiler-rt) cannot link the second.
.PHONY: lint
lint: image ## Check the C++ demos: Clang's warnings as errors, then clang-tidy (.clang-tidy)
	$(CONTAINER_CMD) run --rm $(PODMAN_RUN_FLAGS) \
		--entrypoint /bin/bash \
		$(FILES_TO_MOUNT) \
		$(CONTAINER_NAME) \
		$(REPO_MOUNT)/tools/lint_cpp.sh

.PHONY: sanitize
sanitize: image ## Run the C++ demos under AddressSanitizer and UndefinedBehaviorSanitizer: [DEMO=chapt01/block]
	$(CONTAINER_CMD) run --rm $(PODMAN_RUN_FLAGS) \
		--entrypoint /bin/bash \
		$(FILES_TO_MOUNT) \
		$(CONTAINER_NAME) \
		$(REPO_MOUNT)/tools/sanitize_demos.sh $(DEMO)

# The annotate-every-binding checker (the rule ty cannot enforce). ty itself is not a gate for this port: its
# diagnostics are glfw and imgui stub friction (python/README.md, "Gates").
.PHONY: type-check
type-check: image ## Check that every binding in the Python port is annotated
	$(CONTAINER_CMD) run --rm $(PODMAN_RUN_FLAGS) \
		--entrypoint /bin/bash \
		$(FILES_TO_MOUNT) \
		$(CONTAINER_NAME) \
		/usr/local/bin/shell.sh -c 'cd $(REPO_MOUNT) && exec python tools/check_local_annotations.py --include-module python'

# Local only: tools/ci_local.py reads .github/workflows each run, so a new CI job needs no change here. The macOS and
# Windows job cannot run here and is reported as NOT RUN. CACHED=1 reuses the layer cache.
.PHONY: ci-local
ci-local: ## (local only) Run the CI jobs' make commands, the image built fresh (CACHED=1 reuses the cache)
	python3 tools/ci_local.py $(if $(filter 1,$(CACHED)),--cached)

.PHONY: update-pins
update-pins: ## Re-resolve python/constraints.txt from python/requirements.txt
	$(REQUIRE_IMAGE)
	$(CONTAINER_CMD) run --rm $(PODMAN_RUN_FLAGS) \
		$(SHELL_RUN_FLAGS) \
		$(CONTAINER_NAME) \
		/usr/local/bin/shell.sh -c 'cd $(REPO_MOUNT) && python3 -m venv /tmp/lock && \
			/tmp/lock/bin/pip install --quiet --disable-pip-version-check -r python/requirements.txt && \
			{ echo "# Generated by make update-pins (pip freeze of a clean venv). Do not edit."; \
			  /tmp/lock/bin/pip freeze --all | grep -v "^pip=="; } > python/constraints.txt'

.PHONY: update-glad
update-glad: ## Regenerate the glad OpenGL loader in examples/src/shared/glad on the host (python3, PyPI): [GLAD_VERSION=2.0.8]
	GLAD_VERSION=$(or $(GLAD_VERSION),2.0.8) tools/update-glad.sh

.PHONY: image-export
image-export: ## Export the OCI image to a timestamped tar in the repo root
	$(CONTAINER_CMD) save $(CONTAINER_NAME) -o $(CONTAINER_NAME)-$(shell date +%m-%d-%Y_%H-%M-%S).tar

.PHONY: image-import
image-import: ## Import an OCI image tar: make image-import FILE=foo.tar
	$(CONTAINER_CMD) load -i $(FILE)

# Lists each target whose line carries a "## description" comment, such as
# "image: ## Build the image". The pattern matches a target name (letters, digits,
# "_", "-") and a colon, then "## " and the text; awk splits each match at
# ":...## " into the name and the description.
.PHONY: help
help:
	@grep --extended-regexp '^[a-zA-Z0-9_-]+:.*?## .*$$' $(MAKEFILE_LIST) | sort | awk 'BEGIN {FS = ":.*?## "}; {printf "\033[36m%-30s\033[0m %s\n", $$1, $$2}'

.PHONY: format-markdown
format-markdown: image ## Rewrap the repo's Markdown to 88 columns (mdformat in the image; .mdformat.toml)
	$(CONTAINER_CMD) run $(PODMAN_RUN_FLAGS) --rm --entrypoint /bin/bash \
		-v $(CURDIR):/markdown:z -w /markdown $(CONTAINER_NAME) \
		entrypoint/format-markdown.sh
