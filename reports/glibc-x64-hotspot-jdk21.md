---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-18 16:07:53 EST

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
| CPU Cores (start) | 47 |
| CPU Cores (end) | 38 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 123 |
| Sample Rate | 2.05/sec |
| Health Score | 128% |
| Threads | 10 |
| Allocations | 73 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 6 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (3 unique values: 38-49 cores)</summary>

```
1797627818 47
1797627823 47
1797627828 47
1797627833 47
1797627838 47
1797627843 47
1797627848 47
1797627853 47
1797627858 47
1797627863 47
1797627868 49
1797627873 49
1797627878 49
1797627883 49
1797627888 49
1797627893 49
1797627898 49
1797627903 49
1797627908 49
1797627913 49
```
</details>

---

