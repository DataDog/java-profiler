---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-10 13:06:01 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 91 |
| Sample Rate | 1.52/sec |
| Health Score | 95% |
| Threads | 10 |
| Allocations | 75 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 9 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1796925522 64
1796925527 64
1796925532 64
1796925537 64
1796925542 64
1796925547 64
1796925552 64
1796925557 64
1796925562 64
1796925567 64
1796925572 64
1796925577 64
1796925582 64
1796925587 64
1796925592 64
1796925597 64
1796925602 64
1796925607 64
1796925612 64
1796925617 64
```
</details>

---

