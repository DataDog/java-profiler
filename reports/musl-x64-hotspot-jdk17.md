---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 10:49:41 EST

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
| CPU Cores (start) | 45 |
| CPU Cores (end) | 47 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1194 |
| Sample Rate | 19.90/sec |
| Health Score | 1244% |
| Threads | 14 |
| Allocations | 872 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1421 |
| Sample Rate | 23.68/sec |
| Health Score | 1480% |
| Threads | 16 |
| Allocations | 873 |

<details>
<summary>CPU Timeline (2 unique values: 45-47 cores)</summary>

```
1796831121 45
1796831126 45
1796831131 45
1796831136 45
1796831141 45
1796831146 45
1796831151 45
1796831156 45
1796831161 45
1796831166 47
1796831171 47
1796831176 47
1796831181 47
1796831186 47
1796831191 47
1796831196 47
1796831201 47
1796831206 47
1796831211 47
1796831216 47
```
</details>

---

