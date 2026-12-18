---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-18 16:11:00 EST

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
| CPU Cores (start) | 46 |
| CPU Cores (end) | 35 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 118 |
| Sample Rate | 1.97/sec |
| Health Score | 123% |
| Threads | 11 |
| Allocations | 72 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 11 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (4 unique values: 35-54 cores)</summary>

```
1797627963 46
1797627968 48
1797627973 48
1797627978 48
1797627983 48
1797627988 48
1797627993 48
1797627998 48
1797628003 48
1797628008 48
1797628013 48
1797628018 48
1797628023 48
1797628028 48
1797628033 48
1797628038 48
1797628043 54
1797628048 54
1797628053 35
1797628058 35
```
</details>

---

