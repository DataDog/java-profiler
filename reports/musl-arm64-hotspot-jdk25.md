---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 21:25:28 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 49 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 81 |
| Sample Rate | 1.35/sec |
| Health Score | 84% |
| Threads | 11 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 7 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (3 unique values: 49-59 cores)</summary>

```
1797473988 59
1797473993 59
1797473998 59
1797474003 59
1797474008 59
1797474013 59
1797474018 59
1797474023 54
1797474028 54
1797474033 54
1797474038 54
1797474043 54
1797474048 54
1797474053 54
1797474058 54
1797474063 54
1797474068 54
1797474073 54
1797474078 54
1797474083 54
```
</details>

---

