---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-03 10:34:00 EST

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
| CPU Cores (start) | 38 |
| CPU Cores (end) | 37 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 123 |
| Sample Rate | 2.05/sec |
| Health Score | 128% |
| Threads | 7 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 8 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (5 unique values: 37-56 cores)</summary>

```
1796311634 38
1796311639 38
1796311644 38
1796311649 38
1796311654 38
1796311659 40
1796311664 40
1796311669 42
1796311674 42
1796311679 56
1796311684 56
1796311689 37
1796311694 37
1796311699 37
1796311704 37
1796311709 37
1796311714 37
1796311719 37
1796311724 37
1796311729 37
```
</details>

---

