---
layout: default
title: musl-x64-hotspot-jdk8
---

## musl-x64-hotspot-jdk8 - ✅ PASS

**Date:** 2026-12-08 13:57:32 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 71 |
| CPU Cores (end) | 82 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1015 |
| Sample Rate | 16.92/sec |
| Health Score | 1058% |
| Threads | 11 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1144 |
| Sample Rate | 19.07/sec |
| Health Score | 1192% |
| Threads | 14 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (3 unique values: 71-82 cores)</summary>

```
1796755983 71
1796755988 71
1796755993 71
1796755998 71
1796756003 71
1796756008 73
1796756013 73
1796756018 73
1796756023 73
1796756028 73
1796756033 82
1796756038 82
1796756043 82
1796756048 82
1796756053 82
1796756058 82
1796756063 82
1796756068 82
1796756073 82
1796756078 82
```
</details>

---

