---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-10 15:37:43 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 74 |
| CPU Cores (end) | 63 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 106 |
| Sample Rate | 1.77/sec |
| Health Score | 111% |
| Threads | 11 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 8 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (4 unique values: 63-76 cores)</summary>

```
1796934777 74
1796934782 74
1796934787 74
1796934792 74
1796934797 76
1796934802 76
1796934807 76
1796934812 76
1796934817 76
1796934822 76
1796934827 76
1796934832 76
1796934837 76
1796934842 76
1796934847 68
1796934852 68
1796934857 68
1796934862 68
1796934867 68
1796934872 68
```
</details>

---

