---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-10 07:39:46 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 56 |
| CPU Cores (end) | 57 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 64 |
| Sample Rate | 1.07/sec |
| Health Score | 67% |
| Threads | 9 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 7 |
| Sample Rate | 0.12/sec |
| Health Score | 8% |
| Threads | 4 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (4 unique values: 56-66 cores)</summary>

```
1796906047 56
1796906052 56
1796906057 56
1796906062 56
1796906067 58
1796906072 58
1796906077 58
1796906082 58
1796906087 58
1796906092 58
1796906097 58
1796906102 58
1796906107 66
1796906112 66
1796906117 66
1796906122 57
1796906127 57
1796906132 57
1796906137 57
1796906142 57
```
</details>

---

