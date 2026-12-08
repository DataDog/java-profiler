---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 05:58:47 EST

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
| CPU Cores (start) | 62 |
| CPU Cores (end) | 57 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 123 |
| Sample Rate | 2.05/sec |
| Health Score | 128% |
| Threads | 11 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 6 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (5 unique values: 57-85 cores)</summary>

```
1796727016 62
1796727021 60
1796727026 60
1796727031 60
1796727036 60
1796727041 60
1796727046 60
1796727051 62
1796727056 62
1796727061 62
1796727066 66
1796727071 66
1796727076 66
1796727081 66
1796727086 85
1796727091 85
1796727096 57
1796727101 57
1796727106 57
1796727111 57
```
</details>

---

