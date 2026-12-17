---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-17 04:21:01 EST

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
| CPU Cores (start) | 47 |
| CPU Cores (end) | 46 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 122 |
| Sample Rate | 2.03/sec |
| Health Score | 127% |
| Threads | 10 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 8 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (5 unique values: 38-49 cores)</summary>

```
1797498977 47
1797498982 47
1797498987 49
1797498992 49
1797498997 47
1797499002 47
1797499007 47
1797499012 47
1797499017 49
1797499022 49
1797499027 49
1797499032 49
1797499037 49
1797499042 49
1797499047 49
1797499052 49
1797499057 49
1797499062 49
1797499067 49
1797499072 40
```
</details>

---

