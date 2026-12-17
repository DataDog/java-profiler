---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-16 20:25:19 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 90 |
| Sample Rate | 1.50/sec |
| Health Score | 94% |
| Threads | 11 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 9 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (3 unique values: 54-64 cores)</summary>

```
1797470541 64
1797470546 64
1797470551 64
1797470556 64
1797470561 64
1797470566 64
1797470571 64
1797470576 64
1797470581 64
1797470586 64
1797470591 64
1797470596 64
1797470601 64
1797470606 64
1797470611 64
1797470616 54
1797470621 54
1797470626 54
1797470631 54
1797470636 54
```
</details>

---

