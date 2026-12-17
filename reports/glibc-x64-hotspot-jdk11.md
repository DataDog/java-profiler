---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 01:10:54 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 96 |
| CPU Cores (end) | 77 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 143 |
| Sample Rate | 2.38/sec |
| Health Score | 149% |
| Threads | 10 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 5 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (3 unique values: 77-96 cores)</summary>

```
1797487674 96
1797487679 96
1797487684 96
1797487689 96
1797487694 96
1797487699 96
1797487704 96
1797487709 96
1797487714 96
1797487719 96
1797487724 96
1797487729 79
1797487734 79
1797487739 77
1797487744 77
1797487749 77
1797487754 77
1797487759 77
1797487764 77
1797487769 77
```
</details>

---

