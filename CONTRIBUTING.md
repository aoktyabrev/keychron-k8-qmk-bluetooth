# Contributing

Start with existing implementations in current upstream branches, commit history,
PRs/issues and relevant forks. Compare compatibility, license, memory, timing
and maintenance cost before choosing reuse, adaptation or a new implementation.
Distinguish inherited code from independently implemented overlapping work.

Keep patches focused and preserve copyright/license notices. Include host tests
and separate source/model evidence from hardware observations. Do not commit
private logs, secrets, factory BIN/EXE images, extracted machine code, disassembly,
virtual environments or build artifacts. Do not weaken Flash safety interlocks.
The tested board is described in README; do not expand hardware claims by analogy.

Before sending a change, run `python tests/k8/run_tests.py` and
`python util/build_k8_production.py` (both must pass without warnings), and add
or update a host test for the behavior you touch. Production has 768 bytes of
spare SRAM beyond the reserved stacks; do not reduce stack reservations or
enlarge buffers without a measured budget. Changes to transport, interrupt
ordering and persistent storage need a hardware check before acceptance.
VIA, MCU deep sleep and migration to current upstream are future work; see
[the roadmap](docs/K8_ROADMAP.md).
