---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 06:37:55 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 68 |
| CPU Cores (end) | 65 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1123 |
| Sample Rate | 18.72/sec |
| Health Score | 1170% |
| Threads | 14 |
| Allocations | 792 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1362 |
| Sample Rate | 22.70/sec |
| Health Score | 1419% |
| Threads | 17 |
| Allocations | 756 |

<details>
<summary>CPU Timeline (2 unique values: 65-68 cores)</summary>

```
1796815880 68
1796815885 68
1796815890 68
1796815895 68
1796815900 68
1796815905 68
1796815910 65
1796815915 65
1796815920 65
1796815925 65
1796815930 65
1796815935 65
1796815940 65
1796815945 65
1796815950 65
1796815955 65
1796815960 65
1796815965 65
1796815970 65
1796815975 65
```
</details>

---

