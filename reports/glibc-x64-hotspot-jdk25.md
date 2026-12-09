---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-08 19:50:07 EST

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
| CPU Cores (start) | 43 |
| CPU Cores (end) | 39 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 68 |
| Sample Rate | 1.13/sec |
| Health Score | 71% |
| Threads | 12 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 7 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (6 unique values: 37-45 cores)</summary>

```
1796777181 43
1796777186 43
1796777191 43
1796777196 43
1796777201 45
1796777206 45
1796777211 45
1796777216 45
1796777221 45
1796777226 45
1796777231 43
1796777236 43
1796777241 43
1796777246 43
1796777251 43
1796777256 43
1796777261 40
1796777266 40
1796777271 42
1796777276 42
```
</details>

---

