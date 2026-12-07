---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-07 06:27:03 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 32 |
| CPU Cores (end) | 43 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 78 |
| Sample Rate | 1.30/sec |
| Health Score | 81% |
| Threads | 11 |
| Allocations | 81 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 7 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (3 unique values: 32-60 cores)</summary>

```
1796642575 32
1796642580 32
1796642585 32
1796642590 32
1796642595 32
1796642600 32
1796642605 32
1796642610 32
1796642615 32
1796642620 32
1796642625 32
1796642630 32
1796642635 32
1796642640 32
1796642645 32
1796642650 32
1796642655 32
1796642660 32
1796642665 32
1796642670 32
```
</details>

---

