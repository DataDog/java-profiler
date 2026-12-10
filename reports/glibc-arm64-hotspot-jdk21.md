---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 10:55:30 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 44 |
| CPU Cores (end) | 25 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 57 |
| Sample Rate | 0.95/sec |
| Health Score | 59% |
| Threads | 13 |
| Allocations | 83 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 9 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (4 unique values: 25-44 cores)</summary>

```
1796917766 44
1796917771 44
1796917776 44
1796917781 44
1796917786 44
1796917791 44
1796917796 44
1796917801 44
1796917806 44
1796917811 43
1796917816 43
1796917821 43
1796917826 43
1796917831 43
1796917836 43
1796917842 29
1796917847 29
1796917852 29
1796917857 29
1796917862 25
```
</details>

---

