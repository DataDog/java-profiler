---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-22 06:43:19 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 27 |
| CPU Cores (end) | 16 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 74 |
| Sample Rate | 1.23/sec |
| Health Score | 77% |
| Threads | 9 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 8 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (3 unique values: 16-44 cores)</summary>

```
1797939494 27
1797939499 27
1797939504 27
1797939509 27
1797939514 27
1797939519 27
1797939524 27
1797939529 27
1797939534 27
1797939539 27
1797939544 27
1797939549 27
1797939554 27
1797939559 27
1797939564 27
1797939569 44
1797939574 44
1797939580 44
1797939585 44
1797939590 44
```
</details>

---

