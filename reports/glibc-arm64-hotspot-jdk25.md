---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 14:21:02 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 46 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 91 |
| Sample Rate | 1.52/sec |
| Health Score | 95% |
| Threads | 9 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 11 |
| Allocations | 24 |

<details>
<summary>CPU Timeline (3 unique values: 46-64 cores)</summary>

```
1796843863 64
1796843868 64
1796843873 64
1796843878 64
1796843883 64
1796843888 64
1796843893 64
1796843898 64
1796843903 64
1796843908 64
1796843913 64
1796843918 64
1796843923 64
1796843928 59
1796843933 59
1796843938 59
1796843943 46
1796843948 46
1796843953 46
1796843958 46
```
</details>

---

