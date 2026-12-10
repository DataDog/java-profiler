---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 13:00:27 EST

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
| CPU Cores (start) | 83 |
| CPU Cores (end) | 76 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 134 |
| Sample Rate | 2.23/sec |
| Health Score | 139% |
| Threads | 11 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 8 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (4 unique values: 72-83 cores)</summary>

```
1796925369 83
1796925374 83
1796925379 83
1796925384 83
1796925389 74
1796925394 74
1796925399 74
1796925404 74
1796925409 72
1796925414 72
1796925419 72
1796925424 74
1796925429 74
1796925434 74
1796925439 74
1796925444 74
1796925449 74
1796925454 74
1796925459 74
1796925464 74
```
</details>

---

