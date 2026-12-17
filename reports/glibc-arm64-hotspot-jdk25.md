---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 21:25:26 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 18 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 91 |
| Sample Rate | 1.52/sec |
| Health Score | 95% |
| Threads | 11 |
| Allocations | 49 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 8 |
| Allocations | 24 |

<details>
<summary>CPU Timeline (2 unique values: 18-30 cores)</summary>

```
1797473998 30
1797474003 30
1797474008 30
1797474013 30
1797474018 30
1797474023 30
1797474028 30
1797474033 30
1797474038 30
1797474043 30
1797474048 30
1797474053 30
1797474058 30
1797474063 30
1797474068 30
1797474073 30
1797474078 30
1797474083 30
1797474088 30
1797474093 18
```
</details>

---

