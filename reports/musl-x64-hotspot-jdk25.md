---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 14:16:01 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 69 |
| CPU Cores (end) | 78 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 85 |
| Sample Rate | 1.42/sec |
| Health Score | 89% |
| Threads | 9 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 7 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (2 unique values: 69-78 cores)</summary>

```
1796843414 69
1796843419 69
1796843424 69
1796843429 69
1796843434 69
1796843439 69
1796843444 69
1796843449 78
1796843454 78
1796843459 78
1796843464 78
1796843469 78
1796843474 78
1796843479 78
1796843484 78
1796843489 78
1796843494 78
1796843499 78
1796843504 78
1796843509 78
```
</details>

---

