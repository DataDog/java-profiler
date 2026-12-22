---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-22 06:01:24 EST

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
| CPU Cores (start) | 39 |
| CPU Cores (end) | 76 |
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
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 9 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (4 unique values: 30-76 cores)</summary>

```
1797936900 39
1797936905 30
1797936910 30
1797936915 30
1797936920 30
1797936925 30
1797936930 30
1797936935 30
1797936940 30
1797936945 30
1797936950 30
1797936955 30
1797936960 30
1797936965 30
1797936970 30
1797936975 30
1797936980 39
1797936985 39
1797936990 67
1797936995 67
```
</details>

---

