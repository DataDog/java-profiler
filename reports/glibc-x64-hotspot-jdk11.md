---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-22 11:16:13 EST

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
| CPU Cores (start) | 45 |
| CPU Cores (end) | 50 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 121 |
| Sample Rate | 2.02/sec |
| Health Score | 126% |
| Threads | 8 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 9 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (3 unique values: 45-52 cores)</summary>

```
1797955888 45
1797955893 45
1797955898 45
1797955903 45
1797955908 45
1797955913 45
1797955918 45
1797955923 45
1797955928 45
1797955933 45
1797955938 45
1797955943 45
1797955948 45
1797955953 45
1797955958 45
1797955963 45
1797955968 52
1797955973 52
1797955978 52
1797955983 52
```
</details>

---

