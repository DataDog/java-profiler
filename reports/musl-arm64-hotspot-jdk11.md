---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-14 11:33:27 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 49 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 106 |
| Sample Rate | 1.77/sec |
| Health Score | 111% |
| Threads | 9 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 36 |
| Sample Rate | 0.60/sec |
| Health Score | 37% |
| Threads | 9 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (3 unique values: 49-59 cores)</summary>

```
1797265631 49
1797265636 49
1797265641 49
1797265646 49
1797265651 49
1797265656 49
1797265661 54
1797265666 54
1797265671 54
1797265676 59
1797265681 59
1797265686 59
1797265691 59
1797265696 59
1797265701 59
1797265706 59
1797265711 59
1797265716 59
1797265721 59
1797265726 59
```
</details>

---

