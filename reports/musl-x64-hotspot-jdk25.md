---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-07 09:04:17 EST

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
| CPU Cores (start) | 91 |
| CPU Cores (end) | 92 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 71 |
| Sample Rate | 1.18/sec |
| Health Score | 74% |
| Threads | 10 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 7 |
| Sample Rate | 0.12/sec |
| Health Score | 8% |
| Threads | 6 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (3 unique values: 89-92 cores)</summary>

```
1796651899 91
1796651904 89
1796651909 89
1796651914 89
1796651919 89
1796651924 89
1796651929 89
1796651934 89
1796651939 89
1796651944 89
1796651949 89
1796651954 89
1796651959 89
1796651964 89
1796651969 91
1796651974 91
1796651979 91
1796651984 91
1796651989 91
1796651994 91
```
</details>

---

