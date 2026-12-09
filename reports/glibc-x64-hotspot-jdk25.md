---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 11:42:55 EST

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
| CPU Cores (start) | 23 |
| CPU Cores (end) | 23 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 78 |
| Sample Rate | 1.30/sec |
| Health Score | 81% |
| Threads | 9 |
| Allocations | 79 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 10 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (2 unique values: 21-23 cores)</summary>

```
1796834243 23
1796834248 23
1796834253 23
1796834258 23
1796834263 23
1796834268 23
1796834273 23
1796834278 23
1796834283 23
1796834288 23
1796834293 23
1796834298 23
1796834303 23
1796834308 23
1796834313 23
1796834318 21
1796834323 21
1796834328 21
1796834333 21
1796834338 21
```
</details>

---

