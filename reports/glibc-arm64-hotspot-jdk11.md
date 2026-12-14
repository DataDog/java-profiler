---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-14 11:33:25 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 54 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 106 |
| Sample Rate | 1.77/sec |
| Health Score | 111% |
| Threads | 11 |
| Allocations | 81 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 7 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (3 unique values: 54-64 cores)</summary>

```
1797265671 64
1797265676 64
1797265681 64
1797265686 64
1797265691 64
1797265696 64
1797265701 64
1797265706 64
1797265711 64
1797265716 64
1797265721 64
1797265726 64
1797265731 64
1797265736 64
1797265741 64
1797265746 64
1797265751 64
1797265756 64
1797265761 59
1797265766 59
```
</details>

---

