---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-07 07:17:31 EST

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
| CPU Cores (start) | 19 |
| CPU Cores (end) | 24 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 84 |
| Sample Rate | 1.40/sec |
| Health Score | 87% |
| Threads | 9 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 5 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (2 unique values: 19-24 cores)</summary>

```
1796645616 19
1796645621 19
1796645626 19
1796645631 19
1796645636 19
1796645641 19
1796645646 19
1796645651 19
1796645657 19
1796645662 19
1796645667 19
1796645672 19
1796645677 19
1796645682 19
1796645687 19
1796645692 19
1796645697 24
1796645702 24
1796645707 24
1796645712 24
```
</details>

---

