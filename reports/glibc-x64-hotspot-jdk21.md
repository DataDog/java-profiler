---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-14 09:13:46 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 56 |
| CPU Cores (end) | 77 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 117 |
| Sample Rate | 1.95/sec |
| Health Score | 122% |
| Threads | 10 |
| Allocations | 76 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 5 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (3 unique values: 52-56 cores)</summary>

```
1797257369 56
1797257374 56
1797257379 56
1797257384 56
1797257389 56
1797257394 52
1797257399 52
1797257404 52
1797257409 52
1797257414 52
1797257419 52
1797257424 52
1797257429 52
1797257434 52
1797257439 52
1797257444 52
1797257449 52
1797257454 52
1797257459 54
1797257464 54
```
</details>

---

