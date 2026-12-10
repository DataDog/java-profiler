---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 14:59:40 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 25 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 100 |
| Sample Rate | 1.67/sec |
| Health Score | 104% |
| Threads | 11 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 11 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (2 unique values: 25-30 cores)</summary>

```
1796932481 25
1796932486 25
1796932491 25
1796932496 25
1796932501 25
1796932506 25
1796932511 25
1796932516 25
1796932521 25
1796932526 25
1796932531 25
1796932536 25
1796932541 25
1796932546 25
1796932551 25
1796932556 25
1796932561 25
1796932566 25
1796932571 25
1796932576 30
```
</details>

---

