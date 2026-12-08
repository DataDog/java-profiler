---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 11:30:59 EST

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
| CPU Cores (start) | 91 |
| CPU Cores (end) | 86 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1392 |
| Sample Rate | 23.20/sec |
| Health Score | 1450% |
| Threads | 14 |
| Allocations | 710 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1658 |
| Sample Rate | 27.63/sec |
| Health Score | 1727% |
| Threads | 19 |
| Allocations | 880 |

<details>
<summary>CPU Timeline (5 unique values: 83-91 cores)</summary>

```
1796747092 91
1796747097 83
1796747102 83
1796747107 83
1796747112 83
1796747117 83
1796747122 83
1796747127 84
1796747132 84
1796747137 84
1796747142 86
1796747147 86
1796747152 86
1796747157 86
1796747162 86
1796747167 86
1796747172 88
1796747177 88
1796747182 88
1796747187 86
```
</details>

---

