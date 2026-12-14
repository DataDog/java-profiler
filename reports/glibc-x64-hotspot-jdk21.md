---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-14 11:19:40 EST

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
| CPU Cores (start) | 28 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 126 |
| Sample Rate | 2.10/sec |
| Health Score | 131% |
| Threads | 9 |
| Allocations | 72 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 10 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (3 unique values: 28-32 cores)</summary>

```
1797264827 28
1797264832 28
1797264837 28
1797264842 28
1797264847 28
1797264852 28
1797264857 30
1797264862 30
1797264868 30
1797264873 30
1797264878 32
1797264883 32
1797264888 32
1797264893 32
1797264898 32
1797264903 32
1797264908 32
1797264913 32
1797264918 32
1797264923 32
```
</details>

---

