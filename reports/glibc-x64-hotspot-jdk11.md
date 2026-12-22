---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-22 14:29:18 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 43 |
| CPU Cores (end) | 60 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 123 |
| Sample Rate | 2.05/sec |
| Health Score | 128% |
| Threads | 9 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 8 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (3 unique values: 43-60 cores)</summary>

```
1797967439 43
1797967444 43
1797967449 43
1797967454 43
1797967459 43
1797967464 43
1797967469 43
1797967474 43
1797967479 43
1797967484 43
1797967489 50
1797967494 50
1797967499 50
1797967504 50
1797967509 50
1797967514 50
1797967519 50
1797967524 50
1797967529 50
1797967534 50
```
</details>

---

