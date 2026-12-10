---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-10 07:44:01 EST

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
| CPU Cores (start) | 67 |
| CPU Cores (end) | 62 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 73 |
| Sample Rate | 1.22/sec |
| Health Score | 76% |
| Threads | 9 |
| Allocations | 36 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 13 |
| Sample Rate | 0.22/sec |
| Health Score | 14% |
| Threads | 8 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (3 unique values: 62-67 cores)</summary>

```
1796906454 67
1796906459 67
1796906464 67
1796906469 67
1796906474 65
1796906479 65
1796906484 65
1796906489 65
1796906494 65
1796906499 62
1796906504 62
1796906509 62
1796906514 62
1796906519 62
1796906524 62
1796906529 62
1796906534 62
1796906539 62
1796906544 62
1796906549 62
```
</details>

---

