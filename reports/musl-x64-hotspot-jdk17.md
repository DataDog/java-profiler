---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 17:27:29 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 53 |
| CPU Cores (end) | 45 |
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
| Allocations | 82 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 5 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (5 unique values: 45-55 cores)</summary>

```
1796855063 53
1796855068 53
1796855073 53
1796855078 55
1796855084 55
1796855089 46
1796855094 46
1796855099 48
1796855104 48
1796855109 48
1796855114 48
1796855119 48
1796855124 48
1796855129 48
1796855134 48
1796855139 48
1796855144 48
1796855149 48
1796855154 48
1796855159 45
```
</details>

---

