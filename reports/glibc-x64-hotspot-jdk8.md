---
layout: default
title: glibc-x64-hotspot-jdk8
---

## glibc-x64-hotspot-jdk8 - ✅ PASS

**Date:** 2026-12-08 13:57:30 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 42 |
| CPU Cores (end) | 43 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1077 |
| Sample Rate | 17.95/sec |
| Health Score | 1122% |
| Threads | 12 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1039 |
| Sample Rate | 17.32/sec |
| Health Score | 1082% |
| Threads | 14 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (4 unique values: 42-47 cores)</summary>

```
1796756012 42
1796756017 47
1796756022 47
1796756027 47
1796756032 47
1796756037 47
1796756042 47
1796756047 47
1796756052 47
1796756057 47
1796756062 47
1796756067 47
1796756072 47
1796756077 47
1796756082 47
1796756087 47
1796756092 47
1796756097 47
1796756102 47
1796756107 45
```
</details>

---

