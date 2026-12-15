---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-15 14:27:12 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 103 |
| Sample Rate | 1.72/sec |
| Health Score | 108% |
| Threads | 10 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 31 |
| Sample Rate | 0.52/sec |
| Health Score | 32% |
| Threads | 9 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (4 unique values: 25-32 cores)</summary>

```
1797362508 30
1797362513 30
1797362518 30
1797362523 30
1797362528 25
1797362533 25
1797362538 25
1797362543 25
1797362548 25
1797362553 25
1797362558 25
1797362563 25
1797362568 25
1797362573 27
1797362578 27
1797362583 27
1797362588 27
1797362593 27
1797362598 27
1797362603 32
```
</details>

---

