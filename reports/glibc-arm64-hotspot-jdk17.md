---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-20 05:52:46 EST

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
| CPU Cores (start) | 25 |
| CPU Cores (end) | 20 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 78 |
| Sample Rate | 1.30/sec |
| Health Score | 81% |
| Threads | 9 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 6 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (3 unique values: 15-25 cores)</summary>

```
1797763766 25
1797763771 25
1797763776 25
1797763781 25
1797763786 25
1797763791 25
1797763796 25
1797763801 25
1797763806 25
1797763811 25
1797763816 25
1797763821 15
1797763826 15
1797763831 15
1797763836 15
1797763841 15
1797763846 15
1797763851 15
1797763856 15
1797763861 15
```
</details>

---

