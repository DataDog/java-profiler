---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 06:00:54 EST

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
| CPU Cores (start) | 85 |
| CPU Cores (end) | 63 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 125 |
| Sample Rate | 2.08/sec |
| Health Score | 130% |
| Threads | 10 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 13 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (3 unique values: 63-85 cores)</summary>

```
1796727474 85
1796727479 85
1796727484 85
1796727489 85
1796727494 85
1796727499 85
1796727504 85
1796727509 85
1796727514 85
1796727519 85
1796727524 85
1796727529 63
1796727534 63
1796727539 65
1796727544 65
1796727549 63
1796727554 63
1796727559 63
1796727564 63
1796727569 63
```
</details>

---

