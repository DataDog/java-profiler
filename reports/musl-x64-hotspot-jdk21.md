---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-21 09:47:13 EST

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
| CPU Cores (start) | 63 |
| CPU Cores (end) | 48 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 119 |
| Sample Rate | 1.98/sec |
| Health Score | 124% |
| Threads | 10 |
| Allocations | 78 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 7 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (5 unique values: 42-63 cores)</summary>

```
1797864119 63
1797864124 63
1797864129 63
1797864134 63
1797864139 42
1797864144 42
1797864149 42
1797864154 42
1797864159 42
1797864164 42
1797864169 42
1797864174 42
1797864179 54
1797864184 54
1797864189 45
1797864194 45
1797864199 45
1797864204 45
1797864209 45
1797864214 45
```
</details>

---

