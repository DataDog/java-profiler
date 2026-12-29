---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-29 18:51:47 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 17 |
| CPU Cores (end) | 37 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 131 |
| Sample Rate | 2.18/sec |
| Health Score | 136% |
| Threads | 9 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 7 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (4 unique values: 16-37 cores)</summary>

```
1798588034 17
1798588040 26
1798588045 26
1798588050 26
1798588055 26
1798588060 26
1798588065 26
1798588070 26
1798588075 26
1798588080 16
1798588085 16
1798588090 37
1798588095 37
1798588100 37
1798588105 37
1798588110 37
1798588115 37
1798588120 37
1798588125 37
1798588130 37
```
</details>

---

