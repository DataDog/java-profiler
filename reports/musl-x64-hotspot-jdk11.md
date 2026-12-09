---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 11:33:21 EST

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
| CPU Cores (end) | 75 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 131 |
| Sample Rate | 2.18/sec |
| Health Score | 136% |
| Threads | 10 |
| Allocations | 34 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 9 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (6 unique values: 64-85 cores)</summary>

```
1796833684 74
1796833689 74
1796833694 74
1796833699 74
1796833704 74
1796833709 76
1796833714 76
1796833719 76
1796833724 76
1796833729 76
1796833734 85
1796833739 85
1796833744 64
1796833749 64
1796833754 66
1796833759 66
1796833764 66
1796833769 75
1796833774 75
1796833779 75
```
</details>

---

