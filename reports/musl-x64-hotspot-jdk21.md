---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 00:03:15 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 38 |
| CPU Cores (end) | 18 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 122 |
| Sample Rate | 2.03/sec |
| Health Score | 127% |
| Threads | 11 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 7 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (3 unique values: 18-71 cores)</summary>

```
1796705935 38
1796705940 71
1796705945 71
1796705950 38
1796705955 38
1796705960 38
1796705965 38
1796705970 38
1796705975 38
1796705980 38
1796705985 38
1796705990 38
1796705995 38
1796706000 38
1796706005 38
1796706010 38
1796706015 38
1796706020 18
1796706025 18
1796706030 18
```
</details>

---

