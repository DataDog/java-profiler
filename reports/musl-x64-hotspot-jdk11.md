---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 07:47:46 EST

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
| CPU Cores (start) | 74 |
| CPU Cores (end) | 69 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 146 |
| Sample Rate | 2.43/sec |
| Health Score | 152% |
| Threads | 11 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 7 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (5 unique values: 69-83 cores)</summary>

```
1796906607 74
1796906612 74
1796906617 74
1796906622 76
1796906627 76
1796906632 76
1796906637 76
1796906642 76
1796906647 74
1796906652 74
1796906657 74
1796906662 83
1796906667 83
1796906672 74
1796906677 74
1796906682 74
1796906687 74
1796906692 74
1796906697 74
1796906702 71
```
</details>

---

