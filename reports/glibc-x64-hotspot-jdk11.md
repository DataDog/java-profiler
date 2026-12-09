---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 06:37:54 EST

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
| CPU Cores (start) | 87 |
| CPU Cores (end) | 82 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1387 |
| Sample Rate | 23.12/sec |
| Health Score | 1445% |
| Threads | 15 |
| Allocations | 779 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1683 |
| Sample Rate | 28.05/sec |
| Health Score | 1753% |
| Threads | 18 |
| Allocations | 729 |

<details>
<summary>CPU Timeline (2 unique values: 82-87 cores)</summary>

```
1796815924 87
1796815929 87
1796815934 87
1796815939 87
1796815944 87
1796815949 87
1796815954 87
1796815959 82
1796815964 82
1796815969 82
1796815974 82
1796815979 82
1796815984 82
1796815989 82
1796815994 82
1796815999 82
1796816004 82
1796816009 82
1796816014 82
1796816019 82
```
</details>

---

