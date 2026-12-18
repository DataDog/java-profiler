<!-- Copyright 2026, Datadog, Inc. -->

# Speedlab Benchmarks

Speedlab measures profiling overhead with the same pinned tracer and workload in
both conditions. The control disables profiling. The measured condition enables
the candidate ddprof. This is not a comparison against the tracer's bundled profiler.

## Pipeline layout

The parent `.gitlab-ci.yml` includes
[`.gitlab/benchmarks/speedlab.yml`](../../.gitlab/benchmarks/speedlab.yml). That
fragment has one manual trigger job per workload. It does not include the Speedlab
project template, so a Speedlab outage or a missing access grant cannot stop
ordinary CI.

| Trigger job | Child config | Metric |
| --- | --- | --- |
| `speedlab-java-profiler-petclinic-load` | `speedlab-child-petclinic-load.yml` | Throughput during load |
| `speedlab-java-profiler-petclinic-startup` | `speedlab-child-petclinic-startup.yml` | Time to HTTP readiness |
| `speedlab-java-profiler-dacapo-tomcat` | `speedlab-child-dacapo-tomcat.yml` | Measured Tomcat iteration time |

Each child config includes
[`.gitlab/benchmarks/speedlab-child.yml`](../../.gitlab/benchmarks/speedlab-child.yml)
and runs one benchmark job:

- GitLab resolves the Speedlab project include when an engineer plays a trigger.
  A broken include or access grant fails that trigger or its child. The trigger's
  `allow_failure: true` keeps the parent pipeline green.
- The job downloads the parent's `build-artifact` archive with
  `needs: pipeline: $PARENT_PIPELINE_ID`. It passes the same variable to Speedlab
  as `SPEEDLAB_SOURCE_PIPELINE_ID`, which Speedlab records as the source pipeline.
  Speedlab cannot cross-check this ID, so keep one variable for both.
- The include `ref` and the checkout `SPEEDLAB_REF` pin the same reviewed full
  Speedlab commit SHA. Bump the two pins together in one reviewed change.
- The suite is a literal in each child config. The job exports the suite, the pin
  and the SDK in `before_script`, so a forwarded or project variable cannot change
  them. The triggers do not forward parent pipeline variables.
- A preflight rejects a missing `version.txt` or JAR before Speedlab allocates a host.
  The job is not interruptible and runs with `CLEANUP: 'true'`.

The trigger jobs appear in the parent `benchmarks` stage of eligible branch push
and web pipelines. This includes branches with no PR. They do not appear for tags,
`release/*`, merge queues, schedules, GitLab merge-request pipelines, or
downstream/JDK pipelines.

## Run and inspect

1. Use an authorized pipeline with a successful `build-artifact` job. Play one
   trigger at a time with no variable overrides. Unplayed triggers do not allocate
   hosts or block ordinary CI. A played trigger's failure does not block the pipeline.
2. Find `version.txt` and the exact unclassified `ddprof-lib/build/libs/ddprof-lib-<version>.jar` in that
   pipeline's `build-artifact` archive. Speedlab rejects missing or invalid
   inputs instead of trying classifiers, Maven snapshots, or bundled ddprof.
   If the archive has expired, use a new successful build of the intended commit.
3. Download the `speedlab-data/` artifact of the child job. Check the source
   project, pipeline and commit in the bundle. The pipeline must be the parent
   pipeline. Compare the recorded profiler SHA-256 to the archived JAR. Check that
   both conditions used the same tracer and produced the expected workload metric.
4. Confirm profiler activity during the measured interval. For startup, verify
   activity before readiness; a patched image alone is not evidence. Check the job
   log for errors from `bp-infra cleanup`. The template ignores its exit status, so a
   failed cleanup does not fail the job, and a clean log does not prove the host is gone.
5. Do not cancel a running benchmark job. If a host was launched and the log shows no
   error-free `bp-infra cleanup`, for example after a timeout, a cancellation, a lost
   runner or a cleanup error, report it to the Speedlab team. Include the child
   pipeline and job IDs, the suite and the start time. Speedlab's scheduled cleanup
   currently limits a leftover host to 8 hours; only Speedlab's AWS account can
   terminate it sooner.

Speedlab accepts only versions of the form `X.Y.Z`, `X.Y.Z-SNAPSHOT` or
`X.Y.Z-<suffix>-SNAPSHOT`, where the suffix uses letters, digits, `.`, `_` and `-`.
`utils/compute-version.sh` derives the suffix from the branch name and changes only
`/` to `_`. A branch name with another character, such as `+`, makes the preflight
fail. Rename the branch to run these jobs.

These jobs do not change Benchmarking Platform jobs or publication. They stage
build bytes on the runner; the host does not use a GitLab credential to fetch
that JAR. See `docs/java-profiler-ci.md` at the pinned
[Speedlab](https://github.com/DataDog/speedlab) revision for activation checks.

## Verify changes without hosts

Run `python3 .gitlab/scripts/tests/test_speedlab.py` locally or use
`shell-unit-tests`. The fixture checks do not invoke Speedlab, GitLab, or AWS.
After a pin bump or a rule change, lint the merged parent configuration for
eligible and excluded pipeline contexts, and lint each child config. Lint and
fixture checks do not establish runner checkout access, SSM access, workload
activation, or host teardown.
