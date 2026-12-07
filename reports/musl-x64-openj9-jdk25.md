---
layout: default
title: musl-x64-openj9-jdk25
---

## musl-x64-openj9-jdk25 - ✅ PASS

**Date:** 2026-12-07 06:27:07 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | openj9 |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 94 |
| CPU Cores (end) | 89 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 546 |
| Sample Rate | 9.10/sec |
| Health Score | 569% |
| Threads | 9 |
| Allocations | 456 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 741 |
| Sample Rate | 12.35/sec |
| Health Score | 772% |
| Threads | 11 |
| Allocations | 544 |

<details>
<summary>CPU Timeline (3 unique values: 89-96 cores)</summary>

```
1796642550 94
1796642555 96
1796642560 96
1796642565 96
1796642570 96
1796642575 96
1796642580 96
1796642585 96
1796642590 96
1796642595 96
1796642600 96
1796642605 96
1796642610 96
1796642615 96
1796642620 96
1796642625 96
1796642630 96
1796642635 96
1796642640 96
1796642645 89
```
</details>

---

