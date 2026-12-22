---
layout: default
title: glibc-arm64-zing-jdk21
---

## glibc-arm64-zing-jdk21 - ✅ PASS

**Date:** 2026-12-22 10:17:49 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | zing |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 46 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 141 |
| Sample Rate | 2.35/sec |
| Health Score | 147% |
| Threads | 9 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 7 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (2 unique values: 46-64 cores)</summary>

```
1797952421 46
1797952426 46
1797952431 46
1797952436 46
1797952441 46
1797952446 46
1797952451 46
1797952456 46
1797952461 46
1797952466 46
1797952471 46
1797952476 46
1797952481 46
1797952486 46
1797952491 46
1797952496 46
1797952501 46
1797952507 46
1797952512 46
1797952517 46
```
</details>

---

