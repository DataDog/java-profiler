---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 10:49:40 EST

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
| CPU Cores (start) | 75 |
| CPU Cores (end) | 73 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1027 |
| Sample Rate | 17.12/sec |
| Health Score | 1070% |
| Threads | 14 |
| Allocations | 890 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1184 |
| Sample Rate | 19.73/sec |
| Health Score | 1233% |
| Threads | 17 |
| Allocations | 808 |

<details>
<summary>CPU Timeline (3 unique values: 64-75 cores)</summary>

```
1796831189 75
1796831194 75
1796831199 75
1796831204 75
1796831209 75
1796831214 75
1796831219 75
1796831224 75
1796831229 75
1796831234 75
1796831239 64
1796831244 64
1796831249 64
1796831254 64
1796831259 64
1796831264 64
1796831269 73
1796831274 73
1796831279 73
1796831284 73
```
</details>

---

