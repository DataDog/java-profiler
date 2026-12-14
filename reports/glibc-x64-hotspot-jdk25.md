---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-14 09:53:59 EST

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
| CPU Cores (start) | 61 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 78 |
| Sample Rate | 1.30/sec |
| Health Score | 81% |
| Threads | 10 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 10 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (4 unique values: 59-66 cores)</summary>

```
1797259427 61
1797259432 61
1797259437 61
1797259442 61
1797259447 61
1797259452 59
1797259457 59
1797259462 59
1797259467 59
1797259472 59
1797259477 59
1797259482 59
1797259487 59
1797259492 59
1797259497 59
1797259502 59
1797259507 61
1797259512 61
1797259517 61
1797259522 61
```
</details>

---

