---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-08 13:57:30 EST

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
| CPU Cores (start) | 40 |
| CPU Cores (end) | 42 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 937 |
| Sample Rate | 15.62/sec |
| Health Score | 976% |
| Threads | 12 |
| Allocations | 829 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1108 |
| Sample Rate | 18.47/sec |
| Health Score | 1154% |
| Threads | 16 |
| Allocations | 741 |

<details>
<summary>CPU Timeline (2 unique values: 40-42 cores)</summary>

```
1796755933 40
1796755938 40
1796755943 40
1796755948 40
1796755953 40
1796755958 40
1796755963 40
1796755968 40
1796755973 40
1796755978 40
1796755983 40
1796755988 40
1796755993 40
1796755998 40
1796756003 40
1796756008 40
1796756013 40
1796756018 40
1796756023 40
1796756028 40
```
</details>

---

