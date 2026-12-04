FROM registry.fedoraproject.org/fedora:45

# System-package installation lives in per-group scripts (entrypoint/0N-install-*.sh), host-runnable with
# no container runtime. The dnf cache mount, the tsflags sed and keepcache are build plumbing and stay here.
COPY python/requirements.txt python/constraints.txt /tmp/python/

RUN --mount=type=bind,source=entrypoint/01-install-base.sh,target=/usr/local/bin/01-install-base.sh \
    --mount=type=bind,source=entrypoint/02-install-graphics.sh,target=/usr/local/bin/02-install-graphics.sh \
    --mount=type=cache,target=/var/cache/libdnf5 \
    --mount=type=cache,target=/var/lib/dnf \
    sed -i -e "s@tsflags=nodocs@#tsflags=nodocs@g" /etc/dnf/dnf.conf && \
    echo "keepcache=True" >> /etc/dnf/dnf.conf && \
    /usr/local/bin/01-install-base.sh && \
    /usr/local/bin/02-install-graphics.sh

# The Python port's virtual environment (/venv), built from the pinned lock file; the port's source is bind-mounted,
# never baked.
RUN --mount=type=bind,source=entrypoint/03-install-python.sh,target=/usr/local/bin/03-install-python.sh \
    /usr/local/bin/03-install-python.sh /tmp/python/requirements.txt /tmp/python/constraints.txt && \
    rm -r /tmp/python

# The maintainer's shell configuration (prompt, aliases, format on exit), a late layer so editing it rebuilds almost nothing.
COPY entrypoint/dotfiles/ /root/
RUN echo "source ~/.extrabashrc" >> ~/.bashrc

# mdformat, the Markdown formatter `make format-markdown` runs (entrypoint/format-markdown.sh),
# in its own pinned venv: github.com/billsix/runClaudeInContainer
# tasks/reference/soft-line-length.md.
RUN --mount=type=bind,source=entrypoint/install-mdformat.sh,target=/usr/local/bin/install-mdformat.sh \
    --mount=type=bind,source=entrypoint/mdformat-requirements.txt,target=/usr/local/bin/mdformat-requirements.txt \
    /usr/local/bin/install-mdformat.sh
