---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-14 12:10:33 EST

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
| CPU Cores (start) | 55 |
| CPU Cores (end) | 53 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 85 |
| Sample Rate | 1.42/sec |
| Health Score | 89% |
| Threads | 10 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 9 |
| Sample Rate | 0.15/sec |
| Health Score | 9% |
| Threads | 5 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (2 unique values: 53-55 cores)</summary>

```
1797267996 55
1797268001 55
1797268006 55
1797268011 55
1797268016 55
1797268021 55
1797268026 55
1797268031 55
1797268036 55
1797268042 55
1797268047 55
1797268052 55
1797268057 55
1797268062 55
1797268067 55
1797268072 55
1797268077 55
1797268082 53
1797268087 53
1797268092 53
```
</details>

---

