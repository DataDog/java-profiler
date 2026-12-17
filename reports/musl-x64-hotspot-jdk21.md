---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-16 21:23:31 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 96 |
| CPU Cores (end) | 96 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 119 |
| Sample Rate | 1.98/sec |
| Health Score | 124% |
| Threads | 11 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 10 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (2 unique values: 94-96 cores)</summary>

```
1797473847 96
1797473852 96
1797473857 96
1797473862 96
1797473867 96
1797473872 96
1797473877 96
1797473882 96
1797473887 96
1797473892 96
1797473897 96
1797473902 96
1797473907 96
1797473912 96
1797473917 96
1797473922 96
1797473927 96
1797473932 96
1797473937 94
1797473942 94
```
</details>

---

