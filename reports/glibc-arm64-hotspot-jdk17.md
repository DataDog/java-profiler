---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-17 00:05:25 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk17 |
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
| CPU Samples | 96 |
| Sample Rate | 1.60/sec |
| Health Score | 100% |
| Threads | 10 |
| Allocations | 74 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 10 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1797483688 30
1797483693 30
1797483698 30
1797483703 30
1797483708 30
1797483713 30
1797483718 30
1797483723 30
1797483728 30
1797483733 30
1797483738 30
1797483743 30
1797483748 30
1797483753 30
1797483758 30
1797483763 30
1797483768 30
1797483773 30
1797483778 30
1797483783 30
```
</details>

---

