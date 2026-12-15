<!-- Copyright 2026, Datadog, Inc. -->

# Speedlab Benchmarks

Speedlab measures profiling overhead with the same pinned tracer and workload in
both conditions. The control disables profiling. The measured condition enables
the candidate ddprof. This is not a comparison against the tracer's bundled profiler.

## Availability

The parent `.gitlab-ci.yml` includes
[`.gitlab/benchmarks/speedlab.yml`](../../.gitlab/benchmarks/speedlab.yml). That
fragment pins the Speedlab project include `ref` and the checkout `SPEEDLAB_REF`
to the same reviewed full Speedlab commit SHA. Bump the two pins together in one
reviewed change. Each job exports its suite path. A play-time variable cannot
override the checkout pin or the suite.

These jobs appear in the parent `benchmarks` stage of eligible
branch push and web pipelines. They do not appear for tags, `release/*`, merge
queues, schedules, GitLab merge-request pipelines, or downstream/JDK pipelines.

| Manual job | Metric |
| --- | --- |
| `speedlab-java-profiler-petclinic-load` | Throughput during load |
| `speedlab-java-profiler-petclinic-startup` | Time to HTTP readiness |
| `speedlab-java-profiler-dacapo-tomcat` | Measured Tomcat iteration time |

## Run and inspect

1. Use an authorized pipeline with a successful `build-artifact` job. Play one
   job at a time with no variable overrides. Unplayed jobs do not allocate hosts
   or block ordinary CI. A played job's failure does not block the pipeline.
2. Find `version.txt` and the exact unclassified `ddprof-<version>.jar` in that
   pipeline's `build-artifact` archive. Speedlab rejects missing or invalid
   inputs instead of trying classifiers, Maven snapshots, or bundled ddprof.
   If the archive has expired, use a new successful build of the intended commit.
3. Download the `speedlab-data/` job artifact. Check the source project, pipeline
   and commit in the bundle and compare the recorded profiler SHA-256 to the
   archived JAR. Check that both conditions used the same tracer and produced
   the expected workload metric.
4. Confirm profiler activity during the measured interval. For startup, verify
   activity before readiness; a patched image alone is not evidence. Confirm
   the ephemeral host was terminated, including after a failed run.

These jobs do not change Benchmarking Platform jobs or publication. They stage
build bytes on the runner; the host does not use a GitLab credential to fetch
that JAR. See `docs/java-profiler-ci.md` at the pinned
[Speedlab](https://github.com/DataDog/speedlab) revision for activation checks.

## Verify changes without hosts

Run `python3 .gitlab/scripts/tests/test_speedlab.py` locally or use
`shell-unit-tests`. The fixture checks do not invoke Speedlab, GitLab, or AWS.
After a pin bump or a rule change, lint the merged GitLab configuration for
eligible and excluded pipeline contexts. Lint and fixture checks do not establish runner
checkout access, SSM access, workload activation, or host teardown.
