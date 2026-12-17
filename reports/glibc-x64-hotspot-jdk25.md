---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-17 07:33:30 EST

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
| CPU Cores (start) | 34 |
| CPU Cores (end) | 51 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 69 |
| Sample Rate | 1.15/sec |
| Health Score | 72% |
| Threads | 10 |
| Allocations | 45 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 9 |
| Sample Rate | 0.15/sec |
| Health Score | 9% |
| Threads | 6 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (5 unique values: 28-51 cores)</summary>

```
1797510561 34
1797510566 34
1797510571 28
1797510576 28
1797510581 28
1797510586 28
1797510591 28
1797510596 28
1797510601 28
1797510606 28
1797510611 30
1797510616 30
1797510621 32
1797510626 32
1797510631 32
1797510636 30
1797510641 30
1797510646 30
1797510651 30
1797510656 30
```
</details>

---

