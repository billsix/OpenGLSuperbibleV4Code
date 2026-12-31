# Windows does not let `chapt05/shinyjet` run

**Status:** blocked (reported by William Emerison Six <billsix@gmail.com>, 2026-12-31)

**Blocked on:** the output of the two commands under "What to run", on the maintainer's
Windows machine

**Recheck:** ask for that output; only that machine has it.

**Priority:** 6

**Difficulty:** 2

**Created:** 2026-12-31

## BLUF

On the maintainer's Windows machine `chapt05/shinyjet` was refused because Microsoft
"couldn't verify the program", while the other demos tried there ran. Done means the
cause is confirmed, and either the demo runs or `README.md` says in one line what to do.

## Context (read first)

- **Nothing in this repository sets `shinyjet` apart.** `examples/cmake/chapt05.cmake`
  declares it as it does `litjet` and `shadow`: one source file, the same libraries, no
  manifest, no resource file, no signature.
- **Probable cause, not confirmed: Smart App Control** (Windows 11). It asks a Microsoft
  cloud service about each program when it starts, and an unsigned program the service
  cannot judge is blocked. Every demo is unsigned and freshly built, so each gets its
  own answer, which would explain one refusal among many. Microsoft says a single
  program cannot be exempted:
  <https://support.microsoft.com/windows/smart-app-control-faq-285ea03d-fa88-4d56-882e-6698afdb7003>.
- SmartScreen is less likely: it looks at files marked as downloaded, and its window has
  a "Run anyway" button.

## What to run

In PowerShell, after trying `shinyjet` once more:

```powershell
(Get-MpComputerStatus).SmartAppControlState
Get-WinEvent -LogName Microsoft-Windows-CodeIntegrity/Operational -MaxEvents 200 | Where-Object Id -in 3076,3077 | Format-List TimeCreated,Id,Message
```

`On` in the first, and an event 3077 naming `shinyjet.exe` in the second, confirm it.

## What could be done then

1. Build `shinyjet` again (delete the `.exe` first). The new file is judged afresh, so
   it may pass; nothing promises it.
2. Say in `README.md` that Smart App Control may block a demo at random.
3. Turn Smart App Control off on that machine: the maintainer's decision, since it
   lowers the protection of the whole machine and Microsoft's pages disagree on whether
   it can be turned on again without a reset.
4. Sign the demos. This needs a paid certificate or service; not proposed for example
   code that each reader builds.
