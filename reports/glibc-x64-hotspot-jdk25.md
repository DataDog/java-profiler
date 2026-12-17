---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 19:56:54 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 86 |
| CPU Cores (end) | 73 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 73 |
| Sample Rate | 1.22/sec |
| Health Score | 76% |
| Threads | 11 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 10 |
| Sample Rate | 0.17/sec |
| Health Score | 11% |
| Threads | 9 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (4 unique values: 73-96 cores)</summary>

```
1797468828 86
1797468833 86
1797468838 86
1797468843 96
1797468848 96
1797468853 75
1797468858 75
1797468863 75
1797468868 75
1797468873 75
1797468878 75
1797468883 75
1797468888 75
1797468893 75
1797468898 75
1797468903 75
1797468908 75
1797468913 75
1797468918 75
1797468923 75
```
</details>

---

