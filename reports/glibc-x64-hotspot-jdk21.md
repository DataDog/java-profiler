---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-30 11:11:25 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 93 |
| CPU Cores (end) | 74 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 116 |
| Sample Rate | 1.93/sec |
| Health Score | 121% |
| Threads | 9 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 8 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (4 unique values: 74-96 cores)</summary>

```
1798646817 93
1798646822 93
1798646827 96
1798646832 96
1798646837 96
1798646842 96
1798646847 96
1798646852 96
1798646857 92
1798646862 92
1798646867 92
1798646872 92
1798646877 92
1798646883 92
1798646888 92
1798646893 92
1798646898 92
1798646903 92
1798646908 92
1798646913 74
```
</details>

---

