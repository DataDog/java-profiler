---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 06:13:18 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 41 |
| CPU Cores (end) | 46 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 85 |
| Sample Rate | 1.42/sec |
| Health Score | 89% |
| Threads | 11 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 11 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (2 unique values: 41-46 cores)</summary>

```
1796900878 41
1796900883 41
1796900888 41
1796900893 41
1796900898 41
1796900903 41
1796900908 41
1796900913 41
1796900918 41
1796900923 41
1796900928 46
1796900933 46
1796900938 46
1796900943 46
1796900948 46
1796900953 46
1796900958 46
1796900963 46
1796900968 46
1796900973 46
```
</details>

---

