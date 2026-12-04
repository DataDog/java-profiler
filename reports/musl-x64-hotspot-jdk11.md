---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-04 12:49:28 EST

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
| CPU Cores (start) | 57 |
| CPU Cores (end) | 66 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 133 |
| Sample Rate | 2.22/sec |
| Health Score | 139% |
| Threads | 8 |
| Allocations | 43 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 7 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (2 unique values: 57-66 cores)</summary>

```
1796406302 57
1796406307 57
1796406312 57
1796406317 57
1796406322 66
1796406327 66
1796406332 66
1796406337 66
1796406342 66
1796406347 66
1796406352 66
1796406357 66
1796406362 66
1796406367 66
1796406372 66
1796406377 66
1796406382 66
1796406387 66
1796406392 66
1796406397 66
```
</details>

---

