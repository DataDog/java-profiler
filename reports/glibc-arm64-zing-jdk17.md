---
layout: default
title: glibc-arm64-zing-jdk17
---

## glibc-arm64-zing-jdk17 - ✅ PASS

**Date:** 2026-12-10 09:31:15 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | zing |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ⚠️
| Metric | Value |
|--------|-------|
| Status | QUARANTINED |
| CPU Samples | 155 |
| Sample Rate | 2.58/sec |
| Health Score | 161% |
| Threads | 0 |
| Allocations | 75 |

#### Scenario 2: Tracer+Profiler ⚠️
| Metric | Value |
|--------|-------|
| Status | QUARANTINED |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 0 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1796912823 64
1796912828 64
1796912833 64
1796912838 64
1796912843 64
1796912848 64
1796912853 64
1796912858 64
1796912863 64
1796912868 64
1796912873 64
1796912878 64
1796912883 64
1796912888 64
1796912893 64
1796912898 64
1796912903 64
1796912908 64
1796912913 64
1796912918 64
```
</details>

---

