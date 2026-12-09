---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 18:19:37 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 55 |
| CPU Cores (end) | 60 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 120 |
| Sample Rate | 2.00/sec |
| Health Score | 125% |
| Threads | 9 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 8 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (4 unique values: 47-60 cores)</summary>

```
1796858117 55
1796858122 55
1796858127 55
1796858132 47
1796858137 47
1796858142 58
1796858147 58
1796858152 58
1796858157 58
1796858162 58
1796858167 58
1796858172 58
1796858177 58
1796858182 58
1796858187 58
1796858192 58
1796858197 58
1796858202 58
1796858207 58
1796858212 58
```
</details>

---

