---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 00:54:41 EST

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
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 93 |
| Sample Rate | 1.55/sec |
| Health Score | 97% |
| Threads | 9 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 31 |
| Sample Rate | 0.52/sec |
| Health Score | 32% |
| Threads | 8 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1797486652 30
1797486657 30
1797486662 30
1797486667 30
1797486672 30
1797486677 30
1797486682 30
1797486687 30
1797486692 30
1797486697 30
1797486702 30
1797486707 30
1797486712 30
1797486717 30
1797486722 30
1797486727 30
1797486732 30
1797486737 30
1797486742 30
1797486747 30
```
</details>

---

