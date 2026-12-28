---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-28 05:54:45 EST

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
| CPU Cores (start) | 24 |
| CPU Cores (end) | 45 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 134 |
| Sample Rate | 2.23/sec |
| Health Score | 139% |
| Threads | 11 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 33 |
| Sample Rate | 0.55/sec |
| Health Score | 34% |
| Threads | 10 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (4 unique values: 24-54 cores)</summary>

```
1798454988 24
1798454993 24
1798454998 24
1798455003 24
1798455008 24
1798455013 24
1798455018 24
1798455023 24
1798455028 24
1798455033 26
1798455039 26
1798455044 54
1798455049 54
1798455054 54
1798455059 26
1798455064 26
1798455069 45
1798455074 45
1798455079 45
1798455084 45
```
</details>

---

