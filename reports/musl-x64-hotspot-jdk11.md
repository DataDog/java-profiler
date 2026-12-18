---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 23:58:14 EST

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
| CPU Cores (start) | 37 |
| CPU Cores (end) | 76 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 136 |
| Sample Rate | 2.27/sec |
| Health Score | 142% |
| Threads | 11 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 8 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (5 unique values: 37-76 cores)</summary>

```
1797569677 37
1797569682 39
1797569687 39
1797569693 39
1797569698 39
1797569703 39
1797569708 39
1797569713 39
1797569718 39
1797569723 39
1797569728 41
1797569733 41
1797569738 41
1797569743 41
1797569748 41
1797569753 41
1797569758 41
1797569763 41
1797569768 67
1797569773 67
```
</details>

---

