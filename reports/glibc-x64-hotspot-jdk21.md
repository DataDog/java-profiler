---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-16 20:25:20 EST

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
| CPU Cores (start) | 61 |
| CPU Cores (end) | 87 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 109 |
| Sample Rate | 1.82/sec |
| Health Score | 114% |
| Threads | 9 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 12 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (6 unique values: 54-87 cores)</summary>

```
1797470531 61
1797470536 61
1797470541 61
1797470546 54
1797470551 54
1797470556 63
1797470561 63
1797470566 63
1797470571 63
1797470576 63
1797470581 63
1797470586 63
1797470591 63
1797470596 65
1797470601 65
1797470606 65
1797470611 84
1797470616 84
1797470621 84
1797470626 84
```
</details>

---

