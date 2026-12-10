---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 10:55:29 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 101 |
| Sample Rate | 1.68/sec |
| Health Score | 105% |
| Threads | 10 |
| Allocations | 54 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 34 |
| Sample Rate | 0.57/sec |
| Health Score | 36% |
| Threads | 10 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (2 unique values: 59-64 cores)</summary>

```
1796917751 64
1796917756 64
1796917761 64
1796917766 64
1796917771 64
1796917776 64
1796917781 64
1796917786 64
1796917791 64
1796917796 64
1796917801 64
1796917806 64
1796917811 64
1796917816 64
1796917821 64
1796917826 64
1796917831 64
1796917836 64
1796917841 59
1796917846 59
```
</details>

---

