---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 09:43:22 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 74 |
| CPU Cores (end) | 79 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 110 |
| Sample Rate | 1.83/sec |
| Health Score | 114% |
| Threads | 9 |
| Allocations | 43 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 9 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (5 unique values: 73-79 cores)</summary>

```
1796827037 74
1796827042 74
1796827047 74
1796827052 74
1796827057 74
1796827062 74
1796827067 74
1796827072 74
1796827077 76
1796827082 76
1796827087 76
1796827092 73
1796827097 73
1796827102 77
1796827107 77
1796827112 77
1796827117 79
1796827122 79
1796827127 79
1796827132 79
```
</details>

---

