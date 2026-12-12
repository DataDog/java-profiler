---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-12 05:49:56 EST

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
| CPU Cores (start) | 28 |
| CPU Cores (end) | 61 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 124 |
| Sample Rate | 2.07/sec |
| Health Score | 129% |
| Threads | 9 |
| Allocations | 80 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 6 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (3 unique values: 28-61 cores)</summary>

```
1797072344 28
1797072349 28
1797072354 28
1797072359 28
1797072364 28
1797072369 28
1797072374 28
1797072379 28
1797072384 28
1797072389 28
1797072394 28
1797072399 28
1797072404 30
1797072409 30
1797072414 30
1797072419 30
1797072424 30
1797072429 30
1797072434 30
1797072439 30
```
</details>

---

