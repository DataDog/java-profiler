---
description: Run a Gradle build through the wrapper with the full output captured to a timestamped log, and relay only the status and failure extracts
---
Never run `./gradlew` directly. Run the wrapper exactly as:

```
./.claude/commands/build-and-summarize $ARGUMENTS
```

(with no arguments it runs the default task, `build`).

The wrapper runs Gradle with `--console=plain -i`, captures the full output into
`build/logs/<timestamp>-<task>.log`, and prints only the status line. On failure it
extracts the "What went wrong" section and the failing task/test lines.

Rules:
- Relay the wrapper's printed output as-is; never paste the full log into chat.
- On failure, read the full log named in the wrapper's output before grepping for
  anything rarer. If no log path was printed, use the newest `build/logs/*.log`.
