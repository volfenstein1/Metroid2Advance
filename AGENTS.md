# Working on Metroid II GBA

Read the latest entry in [PROJECT_LOG.md](PROJECT_LOG.md), the next checkpoint in
[ROADMAP.md](ROADMAP.md), and the [verification workflow](verification/README.md)
before pursuing another playable checkpoint. Follow these rules for future work.

## Scope and evidence

- Complete the requested checkpoint and its verification. Prefer existing refills
  and equipment. Collect additional upgrades when required for the route or
  requested by the user; explain why an extra detour is necessary.
- Use the World cartridge as the authority. Before exploring unfamiliar branches,
  map the relevant doors, warp destinations, count conditions and collision
  geometry. Do not infer connectivity from adjacent coordinates or lava graphics.
- Record confirmed route facts and unresolved assumptions separately. Preserve
  useful discoveries in the checkpoint documentation so later sessions can reuse
  them instead of rediscovering them.

## Bound exploration

- Before attempting an unresolved obstacle, record its objective, starting
  snapshot, hypothesis and observable success condition in the checkpoint notes.
  After each attempt, record elapsed wall-clock time, result and next decision;
  use the attempt-log format in [verification/README.md](verification/README.md).
- Run uncertain movement in chunks of at most 600 game frames. Longer known
  traversal or intentional animation waits may be recorded explicitly.
- Movement controllers must stop after 120 consecutive frames without improving
  their intended objective, such as best height toward an exit. Oscillation in
  place is not progress. Exclude known transitions, combat and deliberate waits
  from this movement rule.
- After three failed movement variants at the same obstacle, inspect the room,
  collision rules and input mechanics before trying another variant. Do not keep
  extending the timeout or retain 12,000-frame failed loops.
- Track wall-clock time as well as simulated frames. After ten minutes on one
  obstacle without a new confirmed route fact or a successful traversal, review
  the evidence and change the approach. Smaller input chunks must not become an
  unlimited retry loop. Continue independently with map inspection, a targeted
  trace or a previously verified route, and report the change in approach.
- Count retries across snapshot reloads, changed waypoints, controller changes
  and session handoffs at the same obstacle. A partial search result or incidental
  coordinate change is not a successful traversal. After an inspection, record
  the evidence supporting a different approach before resuming attempts. Apply
  the three-failure inspection rule to unsuccessful combat attempts as well.
- Inspect a search or controller result before issuing dependent movement. A
  partial result, stale-position restore or pending door is not the requested
  endpoint; do not queue an exit input on that assumption.
- Reuse a nearby exploration snapshot instead of replaying the entire approach
  for each experiment. Verify its actual position, bank, pose, inventory and count
  after loading; a snapshot filename is not evidence of its contents.

## Record and verify efficiently

- Keep exploration retries separate from the final input recording. Before the
  final suite, remove failed loops and unnecessary waits, then replay the shorter
  recording from its authoritative starting checkpoint. Input changes can alter
  enemy timing, so validate the resulting route and update its frame assertions.
- Repeated-input compression reduces file size, not replay time. Shortening a
  route means removing unnecessary simulated frames while preserving the proof.
- Use focused checks from a validated checkpoint while developing the route.
  A named `check-<checkpoint>` Make target currently reconstructs earlier saves;
  it is not automatically a focused check.
- Run the full `make -C gba -j4 check` suite after the focused check passes and the
  final recordings are stable. Repeat it only for subsequent changes or failures
  that affect its results. Documentation-only edits do not require gameplay tests.
- Final proof must compare independent World and native GBA cores using the
  unmodified `verification/replay.c`, including pixels, state and SRAM cold boots.
  Exploration shortcuts do not establish native correctness.
- Do not overwrite an input file while a replay is reading it. Keep a live test's
  inputs fixed and poll the existing process until it completes.
- For renderer or compiler performance experiments, use isolated native call
  fixtures to compare outputs and cycle costs before a long checkpoint rebuild
  when practical. These artificial fixtures do not establish gameplay correctness.
- When a native change requires a long replay to rebuild checkpoints, export
  validated intermediate states before the unresolved section. Preserve the ROM
  and its checksum with those states. A GBA snapshot contains executable IWRAM;
  never use it as correctness evidence with a different build. Arrange exports
  before starting so a later failure does not force another full reconstruction
  merely to obtain a diagnostic starting point.
- Record elapsed time separately for exploration, focused verification and the
  full suite, so future duration reports identify where the time went.
- Measure durations with a monotonic clock or process timing. Include retries
  and diagnosis in exploration time. Report measured totals and any unmeasured
  time explicitly; do not reconstruct a precise breakdown from game frames.
- In checkpoint reports and unfinished handoffs, state the concrete difficulty,
  what resolved it or remains blocked, and measured time for exploration,
  focused verification and the full suite. Explain substantial avoidable time
  and the change made to prevent repeating it. Keep the report concise and
  distinguish completed verification from checks still pending.
