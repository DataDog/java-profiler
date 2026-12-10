---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 16:12:14 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 51 |
| CPU Cores (end) | 71 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 144 |
| Sample Rate | 2.40/sec |
| Health Score | 150% |
| Threads | 10 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 12 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (3 unique values: 51-68 cores)</summary>

```
1796936850 51
1796936855 59
1796936860 59
1796936865 68
1796936870 68
1796936875 68
1796936880 68
1796936885 68
1796936891 68
1796936896 68
1796936901 68
1796936906 68
1796936911 68
1796936916 68
1796936921 68
1796936926 68
1796936931 68
1796936936 68
1796936941 68
1796936946 68
```
</details>

---

